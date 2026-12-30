#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
using namespace std;
namespace blue {
const array<Plan, 12>& fleet() {
    static const array<Plan, 12> ship{
        {{{"Баркас", "Fishing boat", "Rybárska loď"}, 65, 8, 2, 35, 3, 14, 0},
         {{"Шлюп", "Sloop", "Šalupa"}, 100, 13, 6, 72, 5, 16, 0},
         {{"Драккар", "Longship", "Drakar"}, 124, 14, 8, 90, 6, 10, 0},
         {{"Когг", "Cog", "Koga"}, 142, 7, 5, 112, 8, 46, 0},
         {{"Галера", "Galley", "Galéra"}, 162, 11, 11, 138, 9, 17, 0},
         {{"Каравелла", "Caravel", "Karavela"}, 178, 15, 12, 175, 10, 30, 1},
         {{"Каракка", "Carrack", "Karaka"}, 225, 10, 14, 205, 12, 60, 1},
         {{"Бригантина", "Brigantine", "Brigantína"}, 188, 17, 16, 230, 12, 24, 1},
         {{"Фрегат", "Frigate", "Fregata"}, 260, 16, 21, 310, 15, 28, 2},
         {{"Галеон", "Galleon", "Galeóna"}, 336, 10, 24, 384, 18, 55, 2},
         {{"Транспорт", "Transport", "Transportná loď"}, 202, 9, 7, 195, 11, 86, 1},
         {{"Линейный", "Ship of the line", "Radová loď"}, 432, 8, 32, 545, 24, 42, 3}}};
    return ship;
}
static unsigned wave(unsigned n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16);
}
constexpr int start = 4 * 24 + 11;
static int clamp100(int v) {
    return clamp(v, 0, 100);
}
void Passage::init(unsigned seed) {
    *this = Passage{};
    salt = seed;
    for (int i = 0; i < 240; i++) {
        auto& h = land[i];
        unsigned k = wave(i + seed);
        h.goods = k % 6;
        int row = i / 24, col = i % 24;
        if ((col < 8 || col > 15) && (k % 5 || col == 3 || col == 20)) {
            h.owner = (col > 11 ? 3 : 0) + min(2, row * 3 / 10);
            h.pop = 170 + k % 850;
            h.works = Port | (k % 3 ? Mill : Fort);
            h.wares = 9;
            h.stock = 12;
        }
    }
    funds.fill(240);
    squad.fill(8);
    for (int j = 0; j < 12; j++)
        crew[j] = {j, j % 6, 100, 75 + int(wave(j + seed) % 20), 0};
    x = 11 * 64 + 32;
    z = 4 * 64 + 12;
    heading = 1.570796327;
    land[start] = {6, 460, 100, 0, 15, 10, Port | Yard | Light | Mill, true, true};
    land[start + 1].seen = true;
    stream();
}
Sector Passage::sector(int i) const {
    auto k = wave(salt + i);
    return {i, i % 24 * 64. + 32 + (i == start ? 0 : int(k % 13) - 6),
            i / 24 * 64. + 32 + (i == start ? 0 : int(k / 17 % 11) - 5),
            i == start ? 10. : ((i % 24 < 8 || i % 24 >= 16) ? 15. + k % 7 : 6. + k % 6),
            double(k % 4)};
}
int Passage::cell() const {
    return clamp(int(z / 64), 0, 9) * 24 + clamp(int(x / 64), 0, 23);
}
void Passage::stream() {
    int i = cell();
    if (i == center)
        return;
    center = i;
    erase_if(tiles,
             [i](auto& t) { return abs(i % 24 - t.id % 24) > 3 || abs(i / 24 - t.id / 24) > 3; });
    for (int j = max(0, i / 24 - 3); j <= min(9, i / 24 + 3); j++)
        for (int l = max(0, i % 24 - 3); l <= min(23, i % 24 + 3); l++) {
            int k = j * 24 + l;
            if (none_of(tiles.begin(), tiles.end(), [k](auto& t) { return t.id == k; })) {
                tiles.push_back(sector(k));
                loads++;
            }
            if (abs(l - i % 24) + abs(j - i / 24) <= 1)
                land[k].seen = true;
        }
}
int Passage::shore() const {
    auto t = sector(cell());
    return hypot(x - t.x, z - t.z) <= t.radius + 12 ? t.id : -1;
}
int Passage::hands(int job) const {
    int n = 0;
    for (auto& u : crew)
        if (u.job == job && u.health >= 40)
            n += 1 + u.xp / 60;
    return n;
}
int Passage::morale() const {
    int s = 0;
    for (auto& u : crew)
        s += u.spirit;
    return s / 12;
}
int Passage::rank() const {
    return min(5, renown / 35);
}
double Passage::wind() const {
    return .42 * sin(clock * .061) + .005 * x + z * .007 + days * .27;
}
bool Passage::storm() const {
    return (wave(salt + days / 3 + cell() / 48) % 7 == 0 && days >= 3) || fmod(clock, 90.) > 74;
}
int Passage::price(int i) const {
    auto& h = land[i];
    return 5 + h.goods * 2 + (h.wares < 4 ? 5 : 0) + (storm() ? 2 : 0);
}
bool Passage::valid() const {
    if (kind < 0 || kind >= 12 || scene < 0 || scene > Board || x < 0 || z < 0 || x >= 1536 ||
        z >= 640 ||
        !isfinite(x + z + heading + clock + walkerX + walkerZ + throttle + pace + rest + villain) ||
        clock < 0 || clock > 1e10 || abs(walkerX) > 30 || abs(walkerZ) > 30 ||
        abs(throttle) > 1.01 || order < -1 || order >= 12 || home < -1 || home >= 60 || owned < 1 ||
        owned >= 4096 || !(owned & (1 << kind)) || hull < 0 || hull > fleet()[kind].hp ||
        sails != clamp100(sails) || mast != clamp100(mast) || food < 0 || food > 120 ||
        battle.size() > 100 || ((scene == Fight || scene == Board) != !battle.empty()) ||
        hooked < -1 || hooked >= int(battle.size()) || (scene == Board && hooked <= 0) ||
        officer < 0 || officer >= 12 || guard < 0 || guard > 49 || renown < 0)
        return false;
    for (auto& h : land)
        if (h.owner < -1 || h.owner > 7 || h.pop < 0 || h.pop > 6000 ||
            h.loyal != clamp100(h.loyal) || h.goods < 0 || h.goods > 5 || h.works < 0 ||
            h.works > 31 || h.stock < 0 || h.stock > 200 || h.wares < 0 || h.wares > 200)
            return false;
    for (auto& u : crew)
        if (u.name < 0 || u.name > 11 || u.job < 0 || u.job >= 6 ||
            u.health != clamp100(u.health) || u.spirit != clamp100(u.spirit) || u.xp < 0 ||
            u.xp > 120)
            return false;
    for (auto& b : battle)
        if (b.kind < 0 || b.kind >= 12 || b.side < 0 || b.side > 1 ||
            !isfinite(b.x + b.z + b.course) || b.target < -1 || b.target >= int(battle.size()) ||
            b.hp < 0 || b.hp > fleet()[b.kind].hp || b.canvas != clamp100(b.canvas) ||
            b.mast != clamp100(b.mast))
            return false;
    for (int i = 0; i < 6; i++)
        if (hold[i] < 0 || hold[i] > 100 || funds[i] < 0 || funds[i] > 100000 || squad[i] < 0 ||
            squad[i] > 50)
            return false;
    return true;
}
} // namespace blue
namespace blue {
void Passage::month(Campaign& g, World& w) {
    int m = g.council.months;
    if (order >= 0 && w.elapsed >= ready) {
        owned |= 1 << order;
        order = -1;
    }
    auto& bank = w.states[g.player].gold;
    auto& council = g.council.realm[g.player];
    array<int, 6> ports{};
    for (int i = 0; i < 240; i++) {
        auto& h = land[i];
        if (h.owner < 0)
            continue;
        h.pop = clamp(h.pop + (h.pop < 950 ? 3 : 0) + (h.works & Port ? 2 : 0) -
                          (h.loyal < 32 ? 12 : 1),
                      25, 6000);
        h.stock = min(100, h.stock + 2 + h.pop / 400);
        int lots = min(h.stock / 2, 1 + bool(h.works & Mill) * 4);
        h.stock -= lots * 2;
        h.wares = min(120, h.wares + lots);
        int n = h.works & Port ? min(3 + int(bool(h.works & Light)), h.wares / 3) : 0;
        h.wares -= n;
        if (h.owner < 6) {
            auto& f = funds[h.owner];
            ports[h.owner] += bool(h.works & Port);
            f = min(24000, f + n + h.pop / 500);
            if (m % 6 == 0 && f > 150) {
                for (int k : {Port, Mill, Light, Fort, Yard})
                    if (!(h.works & k)) {
                        h.works |= k;
                        f -= 55;
                        break;
                    }
            }
        } else if (h.owner == 6 && i != start) {
            // Distribute fractional duties across a three-month cycle. A small
            // port exporting one lot must still pay at the lower tax rates.
            int tax = council.laws[0];
            int value = (n * tax + (m + i) % 3) / 3 - (h.works & Fort ? 1 : 0);
            bank = max(0LL, bank + value);
            revenue += value;
            int change = (council.stability >= 50 ? 1 : -1) + (h.works & Light ? 1 : 0) +
                         (h.works & Fort ? 1 : 0) + council.laws[6] / 3 - tax + 1;
            h.loyal = clamp100(h.loyal + change);
            if (h.loyal < 18) {
                h.owner = 7;
                h.loyal = 70;
                independent++;
                council.stability = max(0, council.stability - 4);
                g.note(w, "⚓ " + to_string(i + 241) +
                              " • Independence / Независимость / Nezávislosť");
            }
        }
    }
    for (int a = 0; a < 6; a++) {
        auto& f = funds[a];
        auto& boats = squad[a];
        // Vessels need refits, and richer ports pay increasing administrative costs.
        f = max(0, f - 3 * boats - ports[a] - f / 26);
        if (m % 12 == a && boats > 3)
            boats -= 1 + int(wave(m + a + salt) % 3);
        if (f > 180 && boats < min(50, 5 + ports[a] * 2)) {
            boats++;
            f -= 55;
        }
        if (f == 0)
            boats = max(1, boats - 1);
        if (m % 6 != a || f < 100)
            continue;
        int pick = -1, best = 0;
        for (int i = 0; i < 240; i++) {
            auto& h = land[i];
            if (h.owner != -1 || i == start + 1)
                continue;
            int d = abs(i % 24 - (a < 3 ? 5 : 18)) + abs(i / 24 - (a % 3 * 3 + 1));
            int score = 30 + int(wave(salt + i + m) % 6) - d * 2;
            if (score > best) {
                best = score;
                pick = i;
            }
        }
        if (pick >= 0 && ports[a] < 32 && m > 12 && (wave(m + salt) % 5 == 0)) {
            auto& h = land[pick];
            h.owner = a;
            h.pop = 80;
            h.works = Port;
            f -= 90;
            foundations++;
        } else if (m % 24 == a && boats > 12) {
            int i = wave(salt + m) % 240;
            auto& h = land[i];
            if (h.owner >= 0 && h.owner < 6 && h.owner != a && ports[h.owner] > 5 &&
                boats + int(wave(salt + m + 73) % 12) > squad[h.owner] + (h.works & Fort ? 8 : 4)) {
                squad[h.owner] = max(1, squad[h.owner] - 3);
                h.owner = a;
                boats -= 5;
                h.pop = h.pop * 9 / 10;
                aiWars++;
            }
        }
    }
}
void Passage::muster(int count) {
    battle.clear();
    battle.reserve(100);
    ticks = signals = 0;
    hooked = -1;
    count = clamp(count, 2, 100);
    scene = Fight;
    for (int s = 0; s < 2; s++)
        for (int j = 0; j < (count + s) / 2; j++) {
            int k =
                j == 0 && !s
                    ? kind
                    : int(wave(salt + j + days + s * 3) % (s ? min(12, kind + 3 + rank()) : 12));
            double side = s ? 1 : -1;
            int lane = j % 10;
            Boat b{side * (23. + j / 10 * 13),
                   (lane ? ((lane + 1) / 2) * (lane % 2 ? 10. : -10.) : 0.),
                   s ? 3.14159265 : 0.,
                   k,
                   s,
                   fleet()[k].hp};
            if (!j && !s) {
                b.hp = hull;
                b.mast = mast;
                b.canvas = sails;
            }
            b.reload = (j * 7 + s) % 18;
            battle.push_back(b);
        }
}
// Resolve salvos on a fixed 100 ms clock. Stable indices also identify boarding targets.
void Passage::exchange(Campaign& g, World& w) {
    if (scene != Fight || battle.empty())
        return;
    ticks++;
    array<int, 2> alive{};
    for (int i = 0; i < int(battle.size()); i++) {
        auto& b = battle[i];
        if (b.flash)
            b.flash--;
        if (!b.hp)
            continue;
        alive[b.side]++;
        if (b.reload)
            b.reload--;
        if (b.target < 0 || battle[b.target].hp == 0 || ticks % 9 == i % 9) {
            double best = 1e12;
            b.target = -1;
            for (int j = 0; j < int(battle.size()); j++) {
                auto& e = battle[j];
                if (e.side == b.side || !e.hp)
                    continue;
                double d = (e.x - b.x) * (e.x - b.x) + (e.z - b.z) * (e.z - b.z);
                if (d < best) {
                    best = d;
                    b.target = j;
                }
            }
        }
        if (b.target < 0)
            continue;
        auto& e = battle[b.target];
        auto& spec = fleet()[b.kind];
        double dx = e.x - b.x, dz = e.z - b.z, d = hypot(dx, dz);
        bool press = !b.side && signals == 1;
        bool retreat = !b.side && signals == 2;
        b.course = atan2(dz, dx) + (retreat ? 3.14159 : 0);
        double speed = spec.speed * .035 * (.15 + .005 * b.canvas + .0035 * b.mast);
        if ((d > (press ? 6 : 15) && !retreat) || (retreat && b.x > -65)) {
            b.x = clamp(b.x + speed * cos(b.course), -82., 82.);
            b.z = clamp(b.z + speed * sin(b.course), -55., 55.);
        }
        if (d < 34 && !b.reload) {
            b.reload = 14 + (storm() ? 5 : 0);
            b.flash = 4;
            int damage = spec.guns + int(wave(ticks + salt + i) % 6) +
                         (i == 0 ? hands(3) + g.book.bonus(8) + g.road.skill[quest::Command] / 4 : 0);
            // An adjacent escort takes part of a broadside intended for its flagship.
            // Transfer damage instead of giving the player free extra hit points.
            if (b.target==0 && battle.size()>=50 && signals!=1) {
                for (auto& escort:battle) {
                    if (escort.side || &escort==&e || escort.hp<=0 ||
                        hypot(escort.x-e.x,escort.z-e.z)>17.) continue;
                    int taken=min(escort.hp,damage/3);
                    escort.hp-=taken;
                    damage-=taken;
                    break;
                }
            }
            e.hp = max(0, e.hp - damage);
            if ((i + ticks) % 3 == 0)
                e.canvas = max(0, e.canvas - damage);
            if ((i + ticks) % 5 == 0)
                e.mast = max(0, e.mast - damage);
        }
    }
    auto& flagship = battle[0];
    hull = flagship.hp;
    sails = flagship.canvas;
    mast = flagship.mast;
    if (!alive[1] || !alive[0] || !hull || ticks > 1500) {
        bool win = hull && (!alive[1] || alive[0] > alive[1]);
        if (win) {
            wins++;
            renown += 14;
            g.road.learn(quest::Command, 18);
            w.states[g.player].gold += corsair ? 68 : 34;
            if (corsair) {
                raids++;
                int rival = land[cell()].owner;
                if (rival >= 0 && rival < 6) {
                    funds[rival] = max(0, funds[rival] - 68);
                    squad[rival] = max(1, squad[rival] - 1);
                }
                if (patent <= w.elapsed) {
                    auto& council = g.council.realm[g.player];
                    council.crime = clamp100(council.crime + 6);
                    council.mandate = clamp100(council.mandate - 4);
                }
                g.road.rep = clamp100(g.road.rep + (patent > w.elapsed ? 3 : -9));
            }
        } else {
            guard = max(0, guard - 2);
            hull = max(12, hull);
            for (auto& u : crew)
                u.spirit = max(0, u.spirit - 15);
        }
        int losses = int(battle.size()) / 2 - alive[0];
        guard = max(0, guard - losses);
        scene = Helm;
        battle.clear();
        hooked = -1;
        throttle = 0;
    }
}
bool Passage::act(Campaign& g, World& w, Action action, int arg) {
    auto& cash = w.states[g.player].gold;
    auto& hero = g.road;
    int i = shore();
    auto& h = land[cell()];
    bool dock = i >= 0 && (h.works & Port), own = i >= 0 && h.owner == 6;
    int load = accumulate(hold.begin(), hold.end(), 0);
    if (scene == Shore && i < 0)
        return false;
    if (scene == Board) {
        if (action == Strike && rest <= 0 && hypot(walkerX, walkerZ - villain) < 2.9) {
            rest = .48;
            foe = max(0, foe - 13 - hero.skill[quest::Blade] - rank());
            if (!foe) {
                auto& prize = battle[hooked];
                owned |= 1 << prize.kind;
                prize.hp = 0;
                guard = min(49, guard + 1);
                hero.learn(quest::Blade, 18);
                hero.trophies++;
                renown += 12;
                cash += 40;
                scene = Fight;
                hooked = -1;
            }
            return true;
        }
        if (action != Retreat)
            return false;
    }
    if (scene == Fight || scene == Board) {
        if (action == Retreat) {
            hull = max(12, battle[0].hp - 15);
            sails = battle[0].canvas;
            mast = battle[0].mast;
            scene = Helm;
            hooked = -1;
            battle.clear();
            throttle = 0;
            return true;
        }
        if (action == Patrol && arg >= 0 && arg <= 2) {
            signals = arg;
            return true;
        }
        if (action != Hook || battle[0].target < 0 || hero.health <= 10)
            return false;
        auto& b = battle[0];
        auto& e = battle[b.target];
        if (!e.hp || hypot(b.x - e.x, b.z - e.z) > 19)
            return false;
        hooked = b.target;
        foe = 56 + e.kind * 4;
        walkerX = 0;
        walkerZ = -3;
        villain = 3;
        rest = 0;
        scene = Board;
        return true;
    }
    switch (action) {
    case Build: {
        if (!dock || !(h.works & Yard) || arg < 0 || arg >= 12 || order != -1)
            return false;
        auto& p = fleet()[arg];
        if (owned & (1 << arg)) {
            if (load > p.cargo || hull != fleet()[kind].hp)
                return false;
            kind = arg;
            hull = p.hp;
        } else {
            if (cash < p.price || p.era > g.atlas.nation[g.player].era)
                return false;
            cash -= p.price;
            ready = w.elapsed + p.days;
            order = arg;
        }
        break;
    }
    case Travel:
        if (scene != Helm || arg < 0 || arg >= 240 || !land[arg].seen ||
            !(land[arg].works & Port) || arg == cell() || !dock || food < 4)
            return false;
        {
            auto t = sector(arg);
            x = t.x;
            z = t.z - t.radius - 6;
            throttle = 0;
            food -= 4;
            stream();
        }
        break;
    case Foot:
        if (scene == Helm)
            scene = Deck;
        else if (scene == Deck && walkerZ < -3)
            scene = Cabin;
        else if (scene == Cabin)
            scene = Deck;
        else
            return false;
        walkerX = walkerZ = throttle = 0;
        break;
    case Return:
        if (scene == Helm) {
            if (i < 0)
                return false;
            scene = Shore;
            walkerX = walkerZ = throttle = 0;
        } else
            scene = Helm;
        break;
    case Fish:
        if (catchDay == w.elapsed || food >= 120 || scene != Helm)
            return false;
        catchDay = w.elapsed;
        harvest = 4 + hands(4) + (kind == 0 ? 9 : 0);
        food = min(120, food + harvest);
        break;
    case Settle:
        if (scene != Shore || i < 0 || h.owner != -1 || cash < 100 || food < 12)
            return false;
        h.owner = 6;
        h.pop = 85;
        h.loyal = 76;
        h.works = Port;
        food -= 12;
        cash -= 100;
        foundations++;
        renown += 12;
        break;
    case Improve:
        if (!own || arg < 0 || arg > 4 || (h.works & (1 << arg)) || cash < 55)
            return false;
        h.works |= 1 << arg;
        cash -= 55;
        h.loyal = clamp100(h.loyal + 8);
        break;
    case Buy:
        if (!dock || h.wares < 1 || cash < price(i) || load >= fleet()[kind].cargo)
            return false;
        cash -= price(i);
        h.wares--;
        hold[h.goods]++;
        break;
    case Sell: {
        if (!dock || arg < 0 || arg >= 6 || !hold[arg])
            return false;
        int profit = arg == h.goods ? 3 : 12 + arg * 2 + hero.skill[quest::Barter] / 4;
        if (i == start && arg == 0)
            profit = 3;
        cash += profit;
        hold[arg]--;
        merchants++;
        revenue += profit;
        hero.learn(quest::Barter, 3);
        renown++;
        break;
    }
    case Provision:
        if (!dock || cash < 12 || food > 95)
            return false;
        food += 25;
        cash -= 12;
        break;
    case Licence:
        if (!own || cash < 45 || patent > w.elapsed)
            return false;
        cash -= 45;
        patent = w.elapsed + 120;
        break;
    case Dig:
        if (scene != Shore || h.dug || hypot(walkerX - 3, walkerZ - 3) > 2)
            return false;
        h.dug = true;
        cash += 21 + wave(salt + i) % 65;
        renown += 8;
        hero.learn(quest::Stride, 10);
        break;
    case Attack:
        if (scene != Helm || lastDuel == w.elapsed || hull < 15)
            return false;
        lastDuel = w.elapsed;
        corsair = arg != 0;
        muster(2 + 2 * guard);
        break;
    case Repair:
        if (!dock || cash < 22 || (sails == 100 && mast == 100 && hull == fleet()[kind].hp))
            return false;
        cash -= 22;
        hull = fleet()[kind].hp;
        sails = mast = 100;
        break;
    case Treat:
        if (cash < 8 || arg < 0 || arg >= 12 || crew[arg].health >= 100)
            return false;
        cash -= 8;
        crew[arg].health = clamp100(crew[arg].health + 20 + hands(2) * 5);
        break;
    case Recall:
        if (scene != Helm || (cell() == start && dock))
            return false;
        cash = max(0LL, cash - 32);
        x = 736;
        z = 268;
        stream();
        throttle = 0;
        food = max(food, 14);
        break;
    case Salary:
        if (cash < 18)
            return false;
        cash -= 18;
        for (auto& u : crew)
            u.spirit = clamp100(u.spirit + 16);
        break;
    case Recruit:
        if (!dock || cash < 48 || guard >= 49)
            return false;
        cash -= 48;
        guard++;
        break;
    default:
        return false;
    }
    return true;
}
bool Passage::step(Campaign& g, World& w, double dt, double turn, double ahead) {
    dt = clamp(dt, 0., .1);
    clock += dt;
    rest = max(0., rest - dt);
    if (scene == Fight) {
        pace += dt;
        while (pace >= .1 && scene == Fight) {
            pace -= .1;
            exchange(g, w);
        }
        return false;
    }
    if (scene != Helm) {
        double limit = scene == Shore ? 5. : scene == Cabin ? 2.45 : 2.;
        double length = scene == Shore ? 5. : scene == Cabin ? 2.1 : 5.;
        double X = clamp(walkerX + turn * dt * 4, -limit, limit),
               Z = clamp(walkerZ + ahead * dt * 4, -length, length);
        if (scene != Cabin || abs(X) > 1.3 || Z < .55) {
            walkerX = X;
            walkerZ = Z;
        }
        if (scene == Board) {
            double gap = walkerZ - villain;
            villain += clamp(gap, -dt * 1.65, dt * 1.65);
            if (int((clock - dt) * 1.25) != int(clock * 1.25) && abs(gap) < 1.9 &&
                abs(walkerX) < 1.6) {
                auto& hero = g.road;
                hero.health = max(1, hero.health - 6);
                if (hero.health <= 10) {
                    hero.wound = max(3, hero.wound);
                    act(g, w, Retreat);
                }
            }
        }
        return false;
    }
    heading += turn * dt * (1.15 + .09 * hands(0));
    throttle = clamp(throttle + ahead * dt * .72, -.35, 1.);
    double flow = wind(), breeze = .74 + .25 * cos(flow - heading);
    double speed = throttle * fleet()[kind].speed * breeze * (.13 + .005 * sails + .0037 * mast) *
                   (.75 + .0025 * morale());
    if (kind == 2 || kind == 4)
        speed += throttle * hands(5);
    double drift = abs(throttle) * .94;
    double nx =
        clamp(x + dt * (cos(heading) * speed + drift * sin(z * .09 + clock * .12)), .1, 1535.9);
    double nz = clamp(z + dt * (sin(heading) * speed + drift * cos(x * .08)), .1, 639.9);
    Sector t = sector(int(nz / 64) * 24 + int(nx / 64));
    if (hypot(nx - t.x, nz - t.z) < t.radius + 2) {
        if (abs(speed) > 7)
            hull = max(1, hull - 3);
        throttle = 0;
    } else {
        x = nx;
        z = nz;
    }
    stream();
    if (abs(throttle) > .1 && t.reef > 1 && hypot(nx - t.x - 22, nz - t.z + 17) < 3 && rest <= 0) {
        hull = max(1, hull - (land[cell()].works & Light ? 1 : 6));
        rest = 2;
    }
    if (int((clock - dt) / 6) == int(clock / 6))
        return false;
    days++;
    food = max(0, food - 2);
    if (storm()) {
        sails = max(0, sails - 6);
        mast = max(0, mast - 3);
        hull = max(1, hull - 3);
    } else if (hands(1))
        hull = min(fleet()[kind].hp, hull + 1);
    for (auto& u : crew) {
        auto k = wave(salt + days * 31 + u.name);
        u.health = clamp100(u.health + (food ? hands(2) / 2 : -5) - (k % 29 == 0 ? 28 : 0));
        u.spirit =
            clamp100(u.spirit + (food ? 0 : -9) - (u.health < 40 ? 4 : 0) - (storm() ? 2 : 0));
        if (days % 4 == 0 && u.health >= 40)
            u.xp = min(120, u.xp + 1);
    }
    if (days % 7 == 0) {
        auto& cash = w.states[g.player].gold;
        int pay = 6 + guard / 2;
        if (cash >= pay)
            cash -= pay;
        else
            for (auto& u : crew)
                u.spirit = max(0, u.spirit - 17);
    }
    if (morale() < 24) {
        mutinies++;
        for (auto& u : crew)
            u.spirit = 55;
        hold.fill(0);
        guard /= 2;
        g.council.realm[g.player].stability = max(0, g.council.realm[g.player].stability - 3);
        act(g, w, Recall);
        g.note(w, "⚓ Бунт / Mutiny / Vzbura");
    }
    return true;
}
} // namespace blue
