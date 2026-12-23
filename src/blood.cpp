#include "campaign.hpp"
#include <algorithm>
#include <cmath>
using namespace std;
using namespace blood;

// Court decisions don't draw from the combat or event RNG streams.
static unsigned fate(unsigned n) {
    n ^= n >> 16;
    n *= 0x7feb352d;
    n ^= n >> 15;
    n *= 0x846ca68b;
    return n ^ (n >> 16);
}
void Campaign::kinGrow() {
    rollCall();
    auto& v = bloodline.people;
    while (v.size() < court.size()) {
        int i = int(v.size());
        unsigned roll = fate(key + 3517u * i + 5227);
        Person p;
        p.face = fate(roll);
        p.nature = roll % 6;
        p.goal = (roll / 17) % 4;
        p.strain = roll % 19;
        p.health = 78 + (roll / 53) % 23;
        int a = court[i].parent, b = line.people[i].parent2;
        if (a >= 0 && a < i && b >= 0 && b < i) {
            // Each four-bit feature is inherited as a unit.
            unsigned mask = 0;
            for (int shift = 0; shift < 32; shift += 4)
                if ((roll >> shift) & 1)
                    mask |= 15u << shift;
            mask = (mask | 15u) & ~240u;
            p.face = (v[a].face & mask) | (v[b].face & ~mask);
            if (roll % 3)
                p.nature = v[roll % 2 ? a : b].nature;
        }
        v.push_back(p);
    }
}
void Campaign::kinInit(const World& w, bool imported) {
    kinGrow();
    for (int i = 0; i < int(court.size()); i++)
        if (court[i].spouse > i)
            bond(i, court[i].spouse, 65);
    for (int a = 0; a < 6; a++) {
        int h = line.throne[a];
        if (!imported)
            record(w, a, Crown, h, court[h].name + " принимает клятвы знати.");
        else
            record(w, a, Pact, h, "Открыта летопись. Правит " + court[h].name + ".");
    }
}
void Campaign::record(const World& w, int realm, int kind, int who, string text, int other) {
    auto date = to_string(w.day) + "." + to_string(w.month) + "." + to_string(w.year);
    bloodline.book.push_back({w.elapsed, realm, kind, who, other, line.throne[realm], date, text});
    if (realm == player)
        note(w, rites[kind] + " • " + text);
}
int Campaign::affection(int a, int b) const {
    if (a == b)
        return 100;
    if (a > b)
        swap(a, b);
    for (auto& v : bloodline.bonds)
        if (v.first == a && v.second == b)
            return v.affection;
    return 0;
}
void Campaign::bond(int a, int b, int delta) {
    if (a == b || a < 0 || b < 0)
        return;
    if (a > b)
        swap(a, b);
    for (auto& v : bloodline.bonds)
        if (v.first == a && v.second == b) {
            v.affection = clamp(v.affection + delta, -100, 100);
            return;
        }
    bloodline.bonds.push_back({a, b, clamp(delta, -100, 100)});
}
bool Campaign::related(int a, int b) const {
    auto ancestors = [&](int i) {
        vector<int> v{i};
        for (int d = 0; d < 2; d++) {
            int n = v.size();
            for (int j = 0; j < n; j++)
                for (int parent : {court[v[j]].parent, line.people[v[j]].parent2})
                    if (parent >= 0 && find(v.begin(), v.end(), parent) == v.end())
                        v.push_back(parent);
        }
        return v;
    };
    auto x = ancestors(a), y = ancestors(b);
    for (int i : x)
        if (find(y.begin(), y.end(), i) != y.end())
            return true;
    return false;
}
void Campaign::wedding(const World& w, int i, int j) {
    bond(i, j, 65);
    record(w, court[i].realm, Wedding, i,
           court[i].name + " и " + court[j].name + " обменялись клятвами.", j);
}
bool Campaign::educate(World& w, int a, int i, int school) {
    if (!living(i) || court[i].realm != a || school < 0 || school >= 5 || age(w, i) < 5 ||
        age(w, i) >= 18 || w.states[a].gold < 45)
        return false;
    auto& p = bloodline.people[i];
    if (p.school >= 0)
        return false;
    w.states[a].gold -= 45;
    p.school = school;
    p.graduation = w.elapsed + 180;
    bond(line.throne[a], i, 12);
    record(w, a, Education, i,
           court[i].name + " начинает обучение. Курс «" + schools[school] + "».");
    return true;
}
bool Campaign::meet(World& w, int i, int action) {
    int h = line.throne[player];
    if (!living(i) || i == h || action < 0 || action > 1 || court[i].realm != player)
        return false;
    auto& p = bloodline.people[i];
    if (w.elapsed < p.contact || (!action && w.states[player].gold < 20) ||
        (action && age(w, i) < 18))
        return false;
    p.contact = w.elapsed + 45;
    auto& ruler = bloodline.people[h];
    if (!action) {
        w.states[player].gold -= 20;
        bond(h, i, 35);
        p.strain = max(0, p.strain - 12);
        stress = max(0, stress - 5);
        remember(i, 12, "Личная аудиенция");
    } else {
        bond(h, i, -55);
        remember(i, -30, "Публичное унижение");
        stress = min(100, stress + (ruler.nature == 0 ? 18 : 6));
        p.strain = min(100, p.strain + 22);
        p.claim = min(100, p.claim + 38);
    }
    int v = affection(h, i);
    record(w, player, Pact, h,
           court[h].name + " и " + court[i].name +
               (v <= -40  ? " стали соперниками."
                : v >= 40 ? " укрепили близкие узы."
                          : " встретились в зале совета."),
           i);
    return true;
}
bool Campaign::spy(World& w, int a) {
    if (a < 0 || a >= 6 || bloodline.spy[a] > w.elapsed || w.states[a].gold < 55)
        return false;
    int h = line.throne[a], worst = -1, score = -1;
    for (int i = 0; i < int(court.size()); i++)
        if (living(i) && court[i].realm == a && i != h && age(w, i) >= 18) {
            int risk = bloodline.people[i].claim + 100 - line.people[i].regard;
            if (risk > score) {
                worst = i;
                score = risk;
            }
        }
    if (worst < 0)
        return false;
    w.states[a].gold -= 55;
    bloodline.spy[a] = w.elapsed + 120;
    auto& p = bloodline.people[worst];
    p.claim = max(0, p.claim - 30);
    if (a == player)
        line.threat = max(0, line.threat - 40);
    record(w, a, Secrets, h,
           "Дознаватель следит за двором. Под подозрением " + court[worst].name + ".", worst);
    return true;
}
bool Campaign::challenge(World& w, int a, int rival) {
    if (!living(rival) || court[rival].realm != a || age(w, rival) < 18 ||
        line.throne[a] == rival || bloodline.wars[a].rival >= 0 || !w.states[a].capital)
        return false;
    int land = line.people[rival].land;
    if (!land || w.lands[land - 1].owner != a) {
        int loyalty = 101;
        land = w.states[a].capital;
        for (auto& p : w.lands)
            if (p.owner == a && p.id != w.states[a].capital && p.loyalty < loyalty) {
                land = p.id;
                loyalty = p.loyalty;
            }
    }
    int allies = 0;
    for (int j = 0; j < int(court.size()); j++)
        if (living(j) && court[j].realm == a && j != rival && j != line.throne[a] &&
            age(w, j) >= 18 && (line.people[j].regard < 32 || affection(j, rival) >= 40)) {
            allies++;
            line.people[j].office = -1;
            if (steward == j)
                steward = -1;
            record(w, a, Secrets, j, court[j].name + " переходит на сторону претендента.", rival);
        }
    bloodline.wars[a] = {rival,
                         land,
                         60 + allies * 12 + bloodline.people[rival].claim / 3,
                         68 + troops[a] / 5,
                         0,
                         w.elapsed + 14,
                         0};
    bond(rival, line.throne[a], -65);
    if (a == player) {
        line.conspirator = -1;
        line.threat = 0;
        if (!line.alarm) {
            line.alarm = 4;
            line.herald = court[rival].name + " требует отречения.";
        }
    }
    record(w, a, Rebellion, rival,
           court[rival].name + " поднимает знамя мятежа. Оплот — " + w.lands[land - 1].name + ".",
           line.throne[a]);
    refresh(w);
    return true;
}
bool Campaign::respond(World& w, int a, int order) {
    if (a < 0 || a >= 6 || order < 0 || order > 3)
        return false;
    auto& c = bloodline.wars[a];
    int i = c.rival;
    if (!living(i))
        return false;
    auto& cash = w.states[a].gold;
    if (order == 1 || order == 2) {
        if (c.policy || cash < (order == 1 ? 55 : 80))
            return false;
        cash -= order == 1 ? 55 : 80;
        c.policy = order;
        return true;
    }
    if (order == 0)
        return false;
    int old = line.throne[a];
    c = {};
    bloodline.people[i].claim = 0;
    bloodline.people[old].claim = 0;
    remember(old, -15, "Отречение");
    record(w, a, Peace, i, court[old].name + " уступает трон. Победитель — " + court[i].name + ".",
           old);
    enthrone(w, a, i);
    refresh(w);
    return true;
}
void Campaign::civilDay(World& w, int a) {
    auto& c = bloodline.wars[a];
    int i = c.rival, h = line.throne[a];
    if (i < 0)
        return;
    if (!living(i) || h == i || !w.states[a].capital || w.lands[c.land - 1].owner != a) {
        record(w, a, Peace, h, "Мятеж утратил опору. Дружины расходятся.");
        c = {};
        refresh(w);
        return;
    }
    if (a != player && !c.policy && w.states[a].gold > 160)
        respond(w, a, bloodline.people[h].nature == 0 ? 2 : 1);
    if (c.due > w.elapsed)
        return;
    auto& p = w.lands[c.land - 1];
    unsigned dice = fate(key + 37u * w.elapsed + a);
    int loss = 10 + dice % 10 + (c.policy == 1 ? 16 : 0) + (c.policy == 2 ? 10 : 0) +
               (bloodline.spy[a] > w.elapsed ? 5 : 0) + (ops.army[a].pos == p.id ? 9 : 0);
    int counter = 11 + (dice / 29) % 13 + (p.loyalty < 45 ? 5 : 0) - (c.policy == 2 ? 9 : 0);
    int dead = min(troops[a], max(1, counter / 4));
    troops[a] -= dead;
    sync(a);
    p.loyalty = clamp(p.loyalty + (c.policy == 2 ? 7 : -4), 0, 100);
    c.rebels = max(0, c.rebels - loss);
    c.loyal = max(0, c.loyal - counter);
    c.turn++;
    c.due += 14;
    c.policy = 0;
    record(w, a, Rebellion, h,
           p.name + " • потери " + to_string(dead) + " бойцов. Силы короны " + to_string(c.loyal) +
               ", мятежников " + to_string(c.rebels) + ".",
           i);
    if (c.loyal && c.rebels && c.turn < 6)
        return;
    if (c.loyal < c.rebels) {
        respond(w, a, 3);
        return;
    }
    c = {};
    line.people[i].land = 0;
    line.people[i].office = -1;
    line.people[i].regard = 45;
    bloodline.people[i].claim = 0;
    record(w, a, Peace, h, court[i].name + " слагает оружие и лишается лена.", i);
    refresh(w);
}
void Campaign::kinDay(World& w) {
    for (int a = 0; a < 6; a++)
        civilDay(w, a);
    if (w.elapsed % 30)
        return;
    for (int a = 0; a < 6; a++) {
        if (!w.states[a].capital)
            continue;
        int h = line.throne[a], plotter = -1, child = -1;
        auto& king = bloodline.people[h];
        if (a == player)
            king.strain = stress;
        for (int i = 0; i < int(court.size()); i++) {
            if (!living(i) || court[i].realm != a)
                continue;
            auto& s = line.people[i];
            auto& x = bloodline.people[i];
            int years = age(w, i);
            if (a != player && years >= 5 && years < 18 && x.school < 0 && child < 0)
                child = i;
            int spouse = court[i].spouse;
            if (spouse > i && living(spouse)) {
                auto& partner = bloodline.people[spouse];
                int closeness = x.strain >= 75 || partner.strain >= 75 ? -4
                                : x.nature == partner.nature           ? 3
                                                                       : 1;
                bond(i, spouse, closeness);
            }
            int aim = x.goal == 0   ? court[i].spouse >= 0 || affection(h, i) >= 40
                      : x.goal == 1 ? i == h
                      : x.goal == 2 ? s.land || s.office >= 0
                                    : w.states[a].gold >= 400;
            int risk = (s.illness >= 0 ? 12 : 0) + (bloodline.wars[a].rival >= 0 ? 6 : 0);
            x.strain = clamp(x.strain + risk + (aim ? -3 : 1) - (x.nature == 5 ? 2 : 0) -
                                 (affection(h, i) >= 40 ? 2 : 0),
                             0, 100);
            x.health = clamp(x.health + (s.illness >= 0   ? -13
                                         : x.strain >= 75 ? -4
                                                          : 1),
                             1, max(40, 100 - max(0, years - 45)));
            if (i == h) {
                if (a == player)
                    stress = x.strain;
                continue;
            }
            if (years < 18)
                continue;
            int pressure = (x.goal == 1 ? 5 : 0) + (x.nature == 1 ? 4 : 0) +
                           (s.regard < 35 ? 11 : -10) + (affection(h, i) <= -40 ? 7 : 0);
            x.claim = clamp(x.claim + pressure - (bloodline.spy[a] > w.elapsed ? 12 : 0), 0, 100);
            if (x.claim >= 65 && (plotter < 0 || bloodline.people[plotter].claim < x.claim))
                plotter = i;
        }
        if (a != player) {
            if (child >= 0 && w.states[a].gold > 180)
                educate(w, a, child, (bloodline.people[child].goal + king.nature) % 5);
            if (plotter >= 0 && king.nature == 3)
                spy(w, a);
            if (w.elapsed % 180 == 0 && w.states[a].gold > 340 &&
                bloodline.feasts[a] <= w.elapsed) {
                w.states[a].gold -= 95;
                bloodline.feasts[a] = w.elapsed + 180;
                king.strain = max(0, king.strain - 8);
                for (int j = 0; j < int(court.size()); j++)
                    if (living(j) && court[j].realm == a) {
                        remember(j, 4, "Приглашение на пир");
                        bond(h, j, 10);
                    }
                record(w, a, Banquet, h, court[h].name + " созывает дома за общий стол.");
            }
            if (w.elapsed % 90 == 0) {
                int best = -1, top = -10000;
                for (int j = 0; j < int(court.size()); j++)
                    if (j != h && living(j) && court[j].realm == a) {
                        auto& x = bloodline.people[j];
                        int score = line.people[j].regard + (court[j].parent == h ? 35 : 0) +
                                    (x.school >= 0 && !x.graduation ? 20 : 0) +
                                    (x.nature == king.nature ? 10 : 0) + x.health / 5;
                        if (score > top) {
                            top = score;
                            best = j;
                        }
                    }
                if (best >= 0 && line.choices[a] != best) {
                    int old = next(a);
                    line.choices[a] = best;
                    if (old >= 0 && old != best) {
                        remember(old, -28, "Обход в очереди на трон");
                        bloodline.people[old].claim = min(100, bloodline.people[old].claim + 34);
                    }
                    record(w, a, Pact, best,
                           "Совет признал наследника. Выбор — " + court[best].name + ".");
                }
            }
        }
        if (plotter >= 0 && bloodline.people[plotter].claim >= 85)
            challenge(w, a, plotter);
    }
}
