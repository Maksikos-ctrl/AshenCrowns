#include "campaign.hpp"
#include <algorithm>
#include <cstdlib>
using namespace std;
using namespace crown;
bool crown::District::connected(int t) const {
    if (t < 0 || t >= 121)
        return false;
    for (int k : {-11, -1, 1, 11}) {
        int j = t + k;
        if (j >= 0 && j < 121 && abs(t % 11 - j % 11) < 2 && lots[j].kind == 1)
            return true;
    }
    return false;
}
void Domain::seed() {
    *this = {};
    for (int i = 0; i < 60; i++) {
        auto& l = towns[i].lots;
        for (int k = 0; k < 11; k++)
            l[k * 11 + 5] = l[55 + k] = {1, 0};
        for (int j : {2, 3, 7, 8}) {
            l[j * 11 + 4] = {2 + (i * 3 + j) % 12, 0};
            l[j * 11 + 6] = {2 + (i + j * 2) % 16, 0};
            l[44 + j] = {2 + (i * 2 + j) % 15, 0};
            l[66 + j] = {2 + (i + j) % 6, 0};
        }
        l[49] = {32, 0};
        l[61] = {21, 0};
        l[59] = {26, 0};
    }
    for (int a = 0; a < 6; a++)
        armies[a].men = 0;
}
bool Domain::valid() const {
    for (auto& d : towns) {
        if (d.lots[60].kind != 1)
            return false;
        for (auto& b : d.lots)
            if (b.kind < 0 || b.kind > kinds || b.ready < 0 || b.ready > 10000000)
                return false;
    }
    for (auto& f : armies)
        if (f.target < -1 || f.target >= 120 || f.men < 0 || f.men > 600 || f.peace < 0 ||
            f.due < 0 || f.wins < 0 || f.wins > 1000000)
            return false;
    return battles >= 0 && battles <= 10000000;
}
bool Campaign::buildLot(World& w, int i, int tile, int kind) {
    if (finished || i < 0 || i >= 60 || kind < 1 || kind > kinds || w.lands[i].owner != player)
        return false;
    auto& d = domain.towns[i];
    auto& cash = w.states[player].gold;
    if (!d.connected(tile) || d.lots[tile].kind || cash < cost(kind))
        return false;
    int wood = (kind + 2) / 7;
    if (stock(i, trade::Wood) < wood)
        return false;
    cash -= cost(kind);
    stock(i, trade::Wood) -= wood;
    d.lots[tile] = {kind, w.elapsed + crown::days(kind)};
    if (kind > 1)
        ++oathbook.projects;
    return true;
}
bool Campaign::levyAbroad(World& w, int a) {
    if (a < 0 || a >= 6 || finished)
        return false;
    auto& f = domain.armies[a];
    auto& s = w.states[a];
    if (!s.capital || s.gold < 60 || f.men > 550 || f.target >= 0 ||
        w.lands[s.capital - 1].pop < 1000)
        return false;
    s.gold -= 60;
    w.lands[s.capital - 1].pop -= 50;
    f.men += 50;
    return true;
}
bool Campaign::sortie(World& w, int a, int target) {
    if (a < 0 || a >= 12 || target < 0 || target >= 120 || finished)
        return false;
    auto& c = atlas.coast[target];
    auto& f = domain.armies[a];
    int b = c.master;
    if (b < 0 || a == b || council.bound(a,b) || f.target >= 0 || f.peace > w.elapsed || f.men < 50 ||
        domain.armies[b].peace > w.elapsed)
        return false;
    if (a < 6) {
        auto& s = w.states[a];
        if (b < 6 || !s.capital || s.gold < 35 || !(c.seen & (1 << a)))
            return false;
        s.gold -= 35;
        atlas.nation[a].treaty[b - 6] = atlas.nation[a].favor[b - 6] = 0;
    } else if (target / 20 != a - 6 || b >= 6)
        return false;
    else
        atlas.nation[b].treaty[a - 6] = atlas.nation[b].favor[a - 6] = 0;
    f.target = target;
    f.due = w.elapsed + 35;
    if (a == player || b == player)
        note(w, "Поход за море • " + names18[target] + " • 35 дней");
    return true;
}
void Campaign::frontier(World& w) {
    if (w.day == 1) {
        for (int i = 0; i < 60; i++) {
            auto& p = w.lands[i];
            int income = 0;
            for (auto& l : domain.towns[i].lots) {
                if (l.kind < 2 || !l.ready || l.ready > w.elapsed)
                    continue;
                int group = (l.kind - 2) / 6;
                if (group == 0 && p.pop < 32000)
                    p.pop += 2;
                if (group == 1 || group == 2)
                    income += 1;
                if (group == 3 && w.month % 3 == 0) {
                    auto& v = stock(i, trade::Grain);
                    v = min(100, v + 1);
                }
                if (group == 4 && w.month == 1)
                    p.loyalty = min(100, p.loyalty + 1);
                if (group == 5 && w.month == 1)
                    atlas.nation[p.owner].points = min(2000, atlas.nation[p.owner].points + 3);
                if (group >= 6 && w.month == 1) {
                    auto& v = stock(i, trade::Arms);
                    v = min(100, v + 1);
                }
            }
            w.states[p.owner].gold += min(8, income);
        }
    }
    for (int a = 0; a < 12; a++) {
        auto& f = domain.armies[a];
        if (a < 6 && !w.states[a].capital) {
            f = {};
            f.men = 0;
            continue;
        }
        if (f.target >= 0 && w.elapsed >= f.due) {
            int i = f.target;
            f.target = -1;
            auto& c = atlas.coast[i];
            int b = c.master;
            if (b < 0 || b == a || ((a < 6) == (b < 6)))
                continue;
            auto& enemyForce = domain.armies[b];
            int guard = council.support(b)/2 + enemyForce.men / (enemyForce.target >= 0 ? 3 : 2) + c.people / 45 + 20;
            int power = f.men + (a < 6 ? atlas.nation[a].guns * 21 : 10);
            bool won = power > guard + int((key + w.elapsed * 17u + i * 31u) % 41);
            f.men = max(0, f.men - (won ? guard / 3 : guard / 2) - 5);
            enemyForce.men = max(0, enemyForce.men - power / 4);
            f.peace = enemyForce.peace = w.elapsed + 720;
            domain.battles++;
            if (won) {
                f.wins++;
                c.master = a;
                c.people -= c.people / 12;
            }
            if (a == player || b == player)
                note(w, names18[i] + (won ? " • смена власти" : " • атака отбита"));
        }
        if (w.day != 1 || a == player || f.target >= 0)
            continue;
        if (a >= 6) {
            int home = (a - 6) * 20, base = 0, enemy = -1;
            for (int k = home; k < home + 20; k++) {
                auto& c = atlas.coast[k];
                if (c.master == a)
                    base++;
                if (c.master >= 0 && c.master < 6 &&
                    (!atlas.nation[c.master].treaty[a - 6] ||
                     ((w.year + a) % 23 == 0 && base >= 3)))
                    enemy = k;
            }
            f.men = min(400, f.men + base);
            if (enemy >= 0 && w.month == a - 5 && f.men >= 180 &&
                f.men + 10 > atlas.coast[enemy].people / 45 +
                                 domain.armies[atlas.coast[enemy].master].men / 2 + 20)
                sortie(w, a, enemy);
        } else if (w.month == a + 1 && w.states[a].gold > 650) {
            for (int i = 0; i < 120; i++) {
                auto& c = atlas.coast[i];
                if (c.master < 6 || !(c.seen & (1 << a)) || atlas.nation[a].treaty[c.master - 6] ||
                    !w.states[a].capital)
                    continue;
                if (f.men < 300 ||
                    (f.men < 500 && f.men <= c.people / 45 + domain.armies[c.master].men / 2 + 30))
                    levyAbroad(w, a);
                else
                    sortie(w, a, i);
                break;
            }
        }
    }
}
