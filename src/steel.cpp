#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include "jobs.hpp"
#include <stdexcept>
using namespace std;
namespace forge {
Item design(int slot, int id) {
    if (slot < 0 || slot >= 5 || id < 0 || id >= sizes[slot])
        throw out_of_range("design");
    static const string base[]{"Меч", "Секира", "Пика", "Лук", "Арбалет", "Эспадон"};
    static const string style[]{"дозора", "странника", "следопыта", "Нагорья", "кузни",
                                "рыцаря", "ветра",     "клятвы",    "дракона", "короны"};
    static const string coats[]{"Стёганка", "Бригантина", "Ламелляр", "Кольчуга",
                                "Кираса",   "Чешуя",      "Панцирь",  "Латы"};
    static const string shields[]{"Баклер", "Капля", "Павеза"};
    static const string helms[]{"Шишак", "Салад", "Шапель", "Барбют"};
    static const string mounts[]{"Бурый пони",          "Вельмарский рысак",  "Серый дестрие",
                                 "Скельдский иноходец", "Дурнский тяжеловоз", "Степной скакун",
                                 "Златогрив",           "Вороной Ардена"};
    if (slot == Weapon) {
        int i = id % 10;
        return {base[id / 10] + string(" ") + style[i], 2 + i * 2 / 3, (i * 7) % 11 + 2,
                1 + (i * 3) % 7, 24 + 6 * i + 4 * (id / 10)};
    }
    if (slot == Horse) {
        constexpr int speed[]{4, 13, 9, 16, 6, 21, 17, 12}, mass[]{3, 7, 18, 6, 23, 4, 10, 15};
        return {mounts[id], speed[id], mass[id], (mass[id] + 2) / 3,
                35 + speed[id] * 2 + mass[id] * 2};
    }
    int family = id / 5, level = id % 5;
    string name = slot == Coat ? coats[family] : slot == Shield ? shields[family] : helms[family];
    return {name + " " + style[level], 2 + family + level, 0, 1 + family * 2 + level / 2,
            18 + family * 8 + level * 7};
}
int State::index(int s) const {
    return selected[s] < 0 ? -1 : offset[s] + selected[s];
}
int State::rank() const {
    constexpr int marks[]{0, 15, 40, 80, 140, 225, 330, 480, 670, 900};
    return int(upper_bound(begin(marks), end(marks), merit) - begin(marks)) - 1;
}
string State::title() const {
    static const string names[]{
        "Ополченец", "Воин",        "Ветеран", "Сержант", "Рыцарь",
        "Капитан",   "Командующий", "Генерал", "Маршал",  "Главнокомандующий"};
    return names[rank()];
}
int State::protection(int slot) const {
    int i = index(slot);
    return i < 0 || !durability[i] ? 0 : design(slot, selected[slot]).power + grade[i] - 1;
}
void State::wear(int slot, int loss) {
    int i = index(slot);
    if (i >= 0)
        durability[i] = max(0, durability[i] - loss);
}
void State::defend(bool block, double dt) {
    guard = block ? min(5., guard + dt) : 0;
    chain = max(0., chain - dt);
    if (!chain)
        combo = 0;
    riposte = max(0., riposte - dt);
}
int State::receive(int hit, int incoming, int stance, bool block, int armor) {
    zone = incoming;
    if (block && guard > 0 && guard <= .205 && stance == incoming - 1) {
        riposte = .78;
        parries++;
        merit++;
        lastDamage = 0;
        return 0;
    }
    int slot = incoming == 0 ? Helm : Coat;
    if (block) {
        hit = max(0, hit / 2 - protection(Shield));
        wear(Shield, 4);
    }
    if (hit)
        wear(slot, 2);
    int dealt = max(0, hit + (incoming == 0 && hit ? 3 : 0) - armor - protection(slot));
    if (dealt)
        wounds[incoming] = min(100, wounds[incoming] + dealt);
    lastDamage = dealt;
    return dealt;
}
int State::strike(int gear, int dir, int base, int resistance) {
    int i = index(Weapon);
    bool melee = gear != 3 && gear != 4;
    combo = melee && chain > 0 && lastDir != dir ? min(3, combo + 1) : 1;
    chain = 1.62;
    lastDir = dir;
    int pierce = array<int, 6>{4, 10, 6, 2, 15, 9}[gear];
    if (i >= 0 && selected[Weapon] / 10 == gear && durability[i]) {
        auto d = design(Weapon, selected[Weapon]);
        base += d.power + 2 * (grade[i] - 1);
        pierce += d.penetration;
        wear(Weapon, 2);
    }
    if (riposte && melee) {
        base += 19;
        counters++;
        merit += 2;
        riposte = 0;
    }
    return max(1, base + 6 * (combo - 1) - max(0, resistance - pierce) - wounds[1] / 8);
}
void State::bombard(int machine, int damage, int watch) {
    int k = machine == tactics::Ram ? 3 : target;
    masonry[k] = max(0, masonry[k] - damage);
    if (machine == tactics::Firepot && damage)
        fire[k] = 5;
    auto prev = fire;
    for (int j = 0; j < 7; j++)
        if (prev[j]) {
            masonry[j] = max(0, masonry[j] - 5);
            fire[j] = max(0, prev[j] - 1);
            if (prev[j] == 3)
                for (int n : {j - 1, j + 1})
                    if (n >= 0 && n < 7 && !prev[n] && masonry[n] && ((watch + j + n) % 3))
                        fire[n] = 4;
        }
}
bool State::valid() const {
    for (int i = 0; i < 143; i++)
        if (grade[i] < 0 || grade[i] > 4 || durability[i] < 0 || durability[i] > 100 ||
            (!grade[i] && durability[i]))
            return false;
    for (int i = 0; i < 5; i++)
        if (selected[i] < -1 || selected[i] >= sizes[i] || (selected[i] >= 0 && !grade[index(i)]))
            return false;
    for (int n : wounds)
        if (n < 0 || n > 100)
            return false;
    for (int n : masonry)
        if (n < 0 || n > 100)
            return false;
    for (int n : fire)
        if (n < 0 || n > 5)
            return false;
    for (int n : {merit, nextCamp, parries, counters, lastDamage})
        if (n < 0 || n > 100000000)
            return false;
    for (double n : {chain, guard, riposte, impulse, momentum})
        if (!isfinite(n) || n < 0 || n > 30)
            return false;
    for (auto& a : line)
        if (a.life < 0 || a.life > 100 || a.nerve < 0 || a.nerve > 100 || a.energy < 0 ||
            a.energy > 100 || a.action < 0 || a.action > 3 || a.target < -1 || a.target >= 192 ||
            !(abs(a.forward) <= 1 && abs(a.side) <= 1))
            return false;
    return combo >= 0 && combo <= 3 && abs(double(lastDir)) <= 1 && wind >= 0 && wind <= 2 &&
           zone >= 0 && zone <= 3 && target >= 0 && target < 7;
}
} // namespace forge
bool Campaign::outfit(World& w, int s, int i, int op) {
    if (s < 0 || s >= 5 || i < 0 || i >= forge::sizes[s] || op < 0 || op > 2 ||
        road.mode != quest::Map || b.land || road.captive || road.fallen ||
        atlas.destination >= 0 || atlas.nation[player].aboard)
        return false;
    int k = forge::offset[s] + i;
    int &level = steel.grade[k], &health = steel.durability[k];
    auto& cash = w.states[player].gold;
    auto d = forge::design(s, i);
    if (op == 0) {
        if (!level) {
            if (cash < d.cost)
                return false;
            cash -= d.cost;
            level = 1;
            health = 100;
            road.learn(quest::Craft, 8);
        }
        steel.selected[s] = i;
        int bit = s == 0 ? i / 10 : s == 1 ? 8 : s == 2 ? 6 : s == 3 ? 7 : -1;
        if (bit >= 0) {
            road.bag |= 1 << bit;
            if (s == 0)
                road.gear = bit;
            else
                road.worn |= 1 << bit;
        }
        return true;
    }
    if (!level || s == 4 || (op == 1 && health == 100) || (op == 2 && (level >= 4 || health < 50)))
        return false;
    int cost = op == 1 ? (105 - health) / 6 : level * 22;
    if (cash < cost)
        return false;
    cash -= cost;
    if (op == 2)
        level++;
    health = 100;
    road.learn(quest::Craft, op == 1 ? 4 : 15);
    return true;
}
bool Campaign::muster(World& w, bool tournament) {
    if (road.mode != quest::Map || b.land || road.captive || road.fallen || event >= 0 ||
        finished || atlas.destination >= 0 || atlas.nation[player].aboard)
        return false;
    int home = road.place < 0 ? w.states[player].capital - 1 : road.place;
    if (home < 0 || home >= 60 || w.lands[home].owner != player)
        return false;
    if (tournament) {
        int fee = steel.elite ? 32 : 12;
        if (road.wound > w.elapsed || w.elapsed < road.nextTrial || w.states[player].gold < fee ||
            !adventure(w, quest::Visit, home))
            return false;
        road.room = 3;
        if (!adventure(w, quest::Contest))
            return false;
        road.body.horse = steel.elite;
        return true;
    }
    auto& food = ops.army[player].food;
    int pay = steel.rank() * 2;
    auto& grain = stock(home, trade::Grain);
    if (steel.nextCamp > w.elapsed || grain < 4 || ops.army[player].pos != home + 1)
        return false;
    grain -= 4;
    food = min(60, food + 10 + steel.rank());
    steel.nextCamp = w.elapsed + 7;
    road.health = min(100, road.health + 12);
    for (auto& x : steel.wounds)
        x = max(0, x - 20);
    w.states[player].gold += pay;
    return true;
}
// Resolve opposing vanguards against one immutable snapshot. Only the main thread commits results.
void Campaign::duelLines() {
    auto& prev = steel.line;
    auto next = prev;
    int sides[] = {player, enemy};
    auto think = [&](int side) {
        int us = sides[side], them = sides[1 - side];
        for (int j = 0; j < 3; j++) {
            auto& band = orders.bands[us][j];
            auto& wing = clash.sides[us].wings[j];
            int lane = opponent(us, j);
            if (lane < 0)
                continue;
            auto& foe = orders.bands[them][lane];
            int enemies = min(32, clash.sides[them].wings[lane].count());
            for (int k = 0; k < min(32, wing.count()); ++k) {
                int id = side * 96 + j * 32 + k;
                auto& a = next[id];
                auto& old = prev[id];
                int t = (1 - side) * 96 + lane * 32;
                double best = 1e6;
                // Lateral corrections are bounded by 0.4. Beyond two slots the
                // minimum possible gap already exceeds the nearest candidate.
                int center = clamp(int(round(k+(band.z-foe.z+old.side)/.66)),0,max(0,enemies-1));
                for (int f = max(0,center-2); f < min(enemies,center+3); f++) {
                    double d = abs(foe.z - band.z + (f - k) * .66 + prev[t + f].side - old.side);
                    if (d < best) {
                        best = d;
                        a.target = t + f;
                    }
                }
                if (!enemies)
                    continue;
                auto& rival = prev[a.target];
                bool reach = abs(foe.x - band.x) < 6 && best < 3;
                a.nerve =
                    clamp(wing.morale + int((id * 17 + key) % 19) - 9 - (100 - a.life) / 3, 0, 100);
                a.action = !reach                                            ? 0
                           : a.nerve < 21 || a.life < 18                     ? 3
                           : a.energy < 25 || ((b.step + k + side) % 4 == 0) ? 2
                                                                             : 1;
                a.energy = clamp(a.energy + (a.action == 1 ? -17 : 10), 0, 100);
                if (reach && rival.action == 1)
                    a.life = max(0, a.life - (a.action == 2 ? 2 : 11));
                a.forward = lerp(old.forward, a.action == 3 ? -.7 : a.action == 1 ? .46 : 0., .72);
                a.side = clamp((foe.z - band.z + (a.target - t - k) * .66) * .2, -.4, .4);
            }
        }
    };
    if (b.men[player] + b.men[enemy] >= 1000) {
        auto task = ashen::jobs().submit([&]{think(1);});
        try { think(0); } catch(...) { task.wait(); throw; }
        task.get();
    } else {
        think(0);
        think(1);
    }
    prev = next;
}
