#include "campaign.hpp"
#include <algorithm>
#include <set>
using namespace std;
void Campaign::letter(const World& w, int a, int b, string s) {
    string text = leaders[ruler(a)].name + " → " + leaders[ruler(b)].name + "   •   " + s;
    note(w, text);
    letters.insert(letters.begin(), log.front());
    if (letters.size() > 90)
        letters.pop_back();
}
int Campaign::count(const World& w, int a) const {
    return count_if(w.lands.begin(), w.lands.end(), [a](auto& p) { return p.owner == a; });
}
vector<int> Campaign::options(const World& w) const {
    auto pool = held;
    if (offer == 2)
        for (auto& p : w.lands)
            if (pool.size() < 3 && p.owner == enemy && p.id != w.states[enemy].capital &&
                border(w, player, p.id) && find(pool.begin(), pool.end(), p.id) == pool.end())
                pool.push_back(p.id);
    return pool;
}
bool Campaign::feast(World& w) {
    if (w.elapsed < banquet || w.states[player].gold < 95)
        return false;
    w.states[player].gold -= 95;
    banquet = w.elapsed + 90;
    for (int i : {player * 2, player * 2 + 1})
        trust[i] = min(100, trust[i] + 15);
    stress = max(0, stress - 8);
    for (int i = 0; i < int(court.size()); i++)
        if (living(i) && court[i].realm == player) {
            bond(line.throne[player], i, 10);
            remember(i, 4, "Приглашение на пир");
        }
    record(w, player, blood::Banquet, line.throne[player], "Общий пир примирил оба дома.");
    return true;
}
int Campaign::limit(const World& w) const {
    int n = count(w, enemy);
    return min({int(held.size()), max(1, n - 1),
                offer == 3                                               ? 0
                : offer == 2 || int(held.size()) - int(lost.size()) >= 2 ? 2
                : held.size() > lost.size()                              ? 1
                                                                         : 0});
}
void Campaign::transfer(World& w, int id, int a) {
    auto& p = w.lands.at(id - 1);
    int b = p.owner;
    p.owner = a;
    p.loyalty = 35;
    revision++;
    if (w.states[b].capital == id) {
        int best = 0;
        w.states[b].capital = 0;
        for (auto& q : w.lands)
            if (q.owner == b && q.pop > best) {
                best = q.pop;
                w.states[b].capital = q.id;
            }
    }
    refresh(w);
    note(w, p.name + " • новый владелец — " + w.states[a].name);
}
void Campaign::terms(World& w) {
    if (!war || offer >= 2)
        return;
    int mode = 0;
    if (lost.size() >= 3 || (!lost.empty() && troops[player] * 4 <= ownStart))
        mode = 3;
    else if (held.size() >= 3 || (!held.empty() && (troops[enemy] * 4 <= enemyStart ||
                                                    count(w, enemy) == int(held.size()))))
        mode = 2;
    else if (troops[enemy] * 2 <= enemyStart || w.elapsed - begin >= 120 || held.size() >= 2)
        mode = 1;
    if (mode == 1 && w.elapsed < deadline)
        return;
    if (mode > offer) {
        offer = mode;
        deadline = w.elapsed + 45;
        letter(w, enemy, player,
               mode == 3   ? "Сложите оружие. Мы требуем город."
               : mode == 2 ? "Мы сдаёмся. Назовите ваши условия."
                           : "Предлагаем прекратить войну.");
    }
}
bool Campaign::sign(World& w, vector<int> ids) {
    if (!war || b.land || !report.empty() || int(ids.size()) > limit(w) ||
        set<int>(ids.begin(), ids.end()).size() != ids.size())
        return false;
    auto pool = options(w);
    for (int id : ids)
        if (find(pool.begin(), pool.end(), id) == pool.end())
            return false;
    int cost = ids.empty() && !offer ? peaceCost() : 0;
    if (w.states[player].gold < cost)
        return false;
    w.states[player].gold -= cost;
    w.states[enemy].gold += cost;
    if (offer == 3 && !lost.empty())
        transfer(w, lost.front(), enemy);
    for (int id : ids)
        transfer(w, id, player);
    auto& r = link(player, enemy);
    r.peace = w.elapsed + 180;
    r.opinion = -15;
    for (int side : {player, enemy}) {
        auto& f = ops.army[side];
        if (!f.pos || w.lands[f.pos - 1].owner != side)
            f.pos = w.states[side].capital;
    }
    for (auto& c : ops.columns)
        if ((c.kind == 0 || c.kind == 3) && (c.side == player || c.side == enemy))
            c.route.clear();
    if (second.pos && w.lands[second.pos - 1].owner != player)
        second.pos = w.states[player].capital;
    holyPeace(w, player, !ids.empty());
    holyPeace(w, enemy, offer == 3 && !lost.empty());
    war = false;
    record(w, player, blood::Peace, line.throne[player], "Подписан мир. Война окончена.");
    truce = r.peace;
    offer = 0;
    held.clear();
    lost.clear();
    letter(w, player, enemy, "Договор скреплён. Перемирие на 180 дней.");
    finished = !w.states[player].capital || count(w, player) == 60;
    if (finished)
        report = "Судьба державы решена";
    return true;
}
bool Campaign::busy(int a) const {
    for (int i = 0; i < 6; i++)
        if (i != a && ties[min(i, a) * 6 + max(i, a)].conflict)
            return true;
    return false;
}
bool Campaign::message(World& w, int a, int action) {
    if (a < 0 || a >= 6 || a == player || !w.states[a].capital || (war && a == enemy))
        return false;
    auto& r = link(player, a);
    if (action == 0) {
        if (w.states[player].gold < 55)
            return false;
        w.states[player].gold -= 55;
        w.states[a].gold += 55;
        r.opinion = min(100, r.opinion + 22);
        letter(w, player, a, "Примите дар в знак доброй воли.");
        letter(w, a, player, "Благодарим за серебро.");
    } else if (action == 1) {
        if (r.pact > w.elapsed)
            return false;
        letter(w, player, a, "Предлагаем договор о ненападении.");
        if (r.offer > w.elapsed ||
            r.opinion + (office(2) >= 0 ? 10 : 0) + leaders[hero].skills[0] >= 25) {
            r.pact = w.elapsed + 365;
            r.offer = 0;
            letter(w, a, player, "Согласны. Год без войны.");
        } else
            letter(w, a, player, "У нас пока нет доверия к вам.");
    } else
        return false;
    return true;
}
void Campaign::politics(World& w) {
    if (war) {
        if (offer == 1 && w.elapsed >= deadline) {
            offer = 0;
            deadline = w.elapsed + 45;
            letter(w, enemy, player, "Срок предложения истёк. Война продолжается.");
        }
        terms(w);
    }
    int d = w.elapsed;
    if (d % 30 != 0)
        return;
    aggression(w);
    auto freeSide = [&](int a) {
        return a != player && w.states[a].capital && (!war || enemy != a);
    };
    for (int a = 0; a < 6; a++)
        if (freeSide(a) && troops[a] < clamp(troops[player] + 20, 130, tactics::limit))
            recruit(w, a);
    for (int a = 0; a < 6; a++)
        for (int b = a + 1; b < 6; b++) {
            auto& r = link(a, b);
            if (!r.conflict)
                continue;
            int pa = troops[a] + council.support(a) + leaders[ruler(a)].skills[1] * 3 + w.rng() % 30;
            int pb = troops[b] + council.support(b) + leaders[ruler(b)].skills[1] * 3 + w.rng() % 30;
            if (church.synods[a].holy == b)
                pa += 15;
            if (church.synods[b].holy == a)
                pb += 15;
            // Forces stretched over many provinces need more garrison detachments.
            pa -= max(0, count(w, a) - 10) * 6;
            pb -= max(0, count(w, b) - 10) * 6;
            int win = pa > pb ? a : b, lose = win == a ? b : a;
            record(w, win, blood::Battle, line.throne[win],
                   "Дружина побеждает войско державы «" + w.states[lose].name + "».");
            troops[lose] = max(0, troops[lose] - 49);
            troops[win] = max(0, troops[win] - 21);
            if (troops[lose] <= 50 || d - r.conflict >= 90) {
                int target = 0;
                for (auto& p : w.lands)
                    if (p.owner == lose && border(w, win, p.id) &&
                        (!target || p.loyalty < w.lands[target - 1].loyalty))
                        target = p.id;
                if (target && troops[win] > troops[lose])
                    transfer(w, target, win);
                holyPeace(w, win, true);
                holyPeace(w, lose, false);
                r.conflict = 0;
                r.peace = d + 365;
                r.opinion = -18;
                letter(w, lose, win, "Принимаем условия мира. Снимаем осаду.");
            }
        }
    for (int a = 0; a < 6; a++)
        if (freeSide(a) && !busy(a)) {
            int choice = -1, score = -1000;
            for (int b = 0; b < 6; b++)
                if (a != b && freeSide(b) && !busy(b)) {
                    auto& r = link(a, b);
                    if (council.bound(a,b) || r.pact > d || r.peace > d)
                        continue;
                    bool adj = false;
                    for (auto& p : w.lands)
                        if (p.owner == b && border(w, a, p.id)) {
                            adj = true;
                            break;
                        }
                    int s = troops[a] - troops[b] - council.support(b) - r.opinion + (adj ? 100 : 0) -
                            max(0, count(w, a) - 10) * 10 + (count(w, b) - 10) * 5 -
                            (exchangeHouse.treaties[a * 6 + b] > d ? 65 : 0);
                    auto& courtFaith = church.synods[a];
                    if (courtFaith.rite == church.synods[b].rite)
                        s -= 25;
                    else if (courtFaith.edict == 2)
                        s += 15;
                    if (courtFaith.schisms)
                        s -= 35;
                    if (s > score) {
                        score = s;
                        choice = b;
                    }
                }
            if (choice < 0)
                continue;
            auto& r = link(a, choice);
            if (score >= 70 && troops[a] >= 90 && w.states[a].gold >= 60) {
                w.states[a].gold -= 60;
                r.conflict = d;
                bless(w, a, choice);
                for (int side : {a, choice})
                    for (auto& p : w.lands)
                        if (p.owner == side && border(w, side == a ? choice : a, p.id) &&
                            march(w, side, p.id))
                            break;
                letter(w, a, choice, "Выдвигаем войска к вашей границе.");
            } else if (leaders[ruler(a)].skills[0] >= 8) {
                r.pact = d + 120;
                r.opinion = min(100, r.opinion + 8);
                letter(w, a, choice, "Скрепим мир на четыре месяца.");
            }
        }
    if (d % 90 == 30)
        for (int j = 0; j < 6; j++) {
            int a = (j + d / 90) % 6;
            auto& r = link(player, a);
            if (freeSide(a) && r.pact <= d && r.peace <= d) {
                r.offer = d + 90;
                letter(w, a, player, "Примете пакт на год? Ждём 90 дней.");
                break;
            }
        }
}
void Campaign::founding() {
    trust.fill(55);
    static const string names[] = {"Леон", "Ида",  "Саян",  "Тая", "Финн",  "Сага",
                                   "Реми", "Лена", "Лукас", "Ада", "Вальд", "Элла"};
    for (int a = 0; a < 6; a++) {
        int h = ruler(a), k = h ^ 1, n = court.size();
        court.push_back({leaders[h].name, a, h, -leaders[h].age * 365, h % 2, n + 1});
        court.push_back({leaders[k].name, a, k, -leaders[k].age * 365, k % 2, n});
        court.push_back({names[a * 2], a, h, -7 * 365, 0, -1, n});
        court.push_back({names[a * 2 + 1], a, h, -5 * 365, 1, -1, n});
        court.push_back({names[(2 * a + 4) % 12], a, k, -21 * 365, 0, -1, -1, 1});
        court.push_back({names[(2 * a + 5) % 12], a, k, -19 * 365, 1, -1, -1, 0});
        court[n].birth = 180 + a * 13;
    }
}
bool Campaign::train(World& w, int i, int k) {
    if (i < 0 || i >= int(court.size()) || k < 0 || k > 2)
        return false;
    auto& n = court[i];
    if (!living(i) || n.realm != player || n.due || n.job == k || w.states[player].gold < 40 ||
        w.elapsed - n.born < 5 * 365 || steward == i)
        return false;
    n.job = k;
    n.due = w.elapsed + 90;
    w.states[player].gold -= 40;
    note(w, n.name + " • началось обучение");
    return true;
}
bool Campaign::appoint(World& w, int i) {
    if (i < 0 || i >= int(court.size()))
        return false;
    auto& n = court[i];
    if (!living(i) || n.realm != player || n.due || n.job < 0 || w.elapsed - n.born < 18 * 365)
        return false;
    if (steward == i)
        return false;
    trust[n.house] = min(100, trust[n.house] + 10);
    trust[n.house ^ 1] = max(0, trust[n.house ^ 1] - 12);
    remember(i, 12, "Место при дворе");
    steward = i;
    note(w, n.name + " • назначение в совет");
    return true;
}
bool Campaign::marry(World& w, int i, int j) {
    if (i < 0 || j < 0 || i >= int(court.size()) || j >= int(court.size()))
        return false;
    auto& a = court[i];
    auto& b = court[j];
    if (!living(i) || !living(j) || related(i, j) || a.parent == j || b.parent == i ||
        line.people[i].parent2 == j || line.people[j].parent2 == i ||
        (a.parent >= 0 && (a.parent == b.parent || a.parent == line.people[j].parent2)) ||
        (line.people[i].parent2 >= 0 && (line.people[i].parent2 == b.parent ||
                                         line.people[i].parent2 == line.people[j].parent2)) ||
        a.realm != player || a.realm == b.realm || !w.states[b.realm].capital || a.spouse >= 0 ||
        b.spouse >= 0 || a.sex == b.sex || w.elapsed - max(a.born, b.born) < 18 * 365 ||
        (war && enemy == b.realm) || a.house == b.house || w.states[player].gold < 80)
        return false;
    a.spouse = j;
    b.spouse = i;
    wedding(w, i, j);
    if (age(w, a.sex ? i : j) < 46)
        a.birth = w.elapsed + 280;
    w.states[player].gold -= 80;
    auto& r = link(player, b.realm);
    r.opinion = min(100, r.opinion + 35);
    r.pact = w.elapsed + 365;
    letter(w, player, b.realm, a.name + " и " + b.name + " соединяют наши дома.");
    return true;
}
void Campaign::family(World& w) {
    if (steward >= 0 && w.elapsed % 90 == 0) {
        int h = court[steward].house ^ 1;
        trust[h] = max(0, trust[h] - 6);
        if (trust[h] < 30) {
            stress = min(100, stress + 8);
            note(w, houses[h] + " • обида на фаворита, стресс +8");
        }
    }

    static const string names[] = {"Эрн",  "Тира", "Дан", "Лея",  "Одрик", "Эмма",
                                   "Ивен", "Ари",  "Рой", "Нора", "Эрик",  "Ина"};
    for (int i = 0, n = court.size(); i < n; i++) {
        auto& a = court[i];
        if (!living(i) || !w.states[a.realm].capital)
            continue;
        auto& pupil = bloodline.people[i];
        if (pupil.graduation && pupil.graduation <= w.elapsed) {
            pupil.graduation = 0;
            remember(i, 9, "Окончил обучение");
            if (i == line.throne[a.realm]) {
                auto& skill = leaders[ruler(a.realm)].skills[pupil.school];
                skill = min(20, skill + 3);
            }
            record(w, a.realm, blood::Education, i,
                   a.name + " завершает курс «" + schools[pupil.school] + "».");
        }
        if (a.due && w.elapsed >= a.due) {
            a.due = 0;
            note(w, a.name + " • ремесло освоено");
        }
        if (a.birth && w.elapsed >= a.birth) {
            int k = w.rng() % 12;
            Noble child{names[k], a.realm, a.house, w.elapsed, k % 2, -1, i};
            a.birth = 0;
            note(w, houses[a.house] + " • родился ребёнок — " + child.name);
            court.push_back(child);
            growLine();
            int baby = int(court.size()) - 1;
            bond(i, baby, 32);
            bond(line.people[baby].parent2, baby, 32);
            record(w, child.realm, blood::Birth, baby,
                   "В доме «" + houses[child.house] + "» родился ребёнок — " + child.name + ".", i);
        }
    }
}
